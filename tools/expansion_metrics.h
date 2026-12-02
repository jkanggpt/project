/* expansion_metrics.h — 무창 검사의 일별 상태와 사건 진단 CSV */
#ifndef CASTLE_EXPANSION_METRICS_H
#define CASTLE_EXPANSION_METRICS_H
#include "entity.h" /* entity.h의 선언을 이용함 */
#include "expansion.h"
#include "platform.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <stdio.h>
typedef struct MetricContext {
    FILE *events; /* 파일 스트림(events) 저장 공간을 선언함 */
    World *world;
    int day, pop, rank, research, no_progress;
    FILE *immigration, *promotion, *habitats, *people, *prices, *hubs; /* 파일 스트림(immigration)·승급(promotion)·habitats·주민들(people)·가격목록(prices)·hubs 저장 공간을 선언함 */
    FILE *animals, *production, *workers, *raids;
} MetricContext;
static int metric_open_details(MetricContext *ctx, const char *out, int difficulty, int seed) { /* metric 열기 details 관련 처리를 수행함 */
    static const char *const names[] = {"immigration", "promotion", "habitats",   "people",  "prices",
                                        "hubs",        "animals",   "production", "workers", "raids"};
    static const char *const headers[] = { /* static const char *const headers[]: 배열·구조체 초기 항목을 지정함 */
        "day,last_arrival_day,cooldown_remaining,next_check_day,is_eligible,all_rejection_reasons,status,"
        "group_size,arrival_type,permanent_pop_before_arrivals_estimate,permanent_pop_after,special_waves,"
        "refill_day\n", /* headers의 순서에 맞춰 "refill_day\n" 초기 데이터를 배치함 */
        "day,target_rank,lacks_population,lacks_happiness,lacks_valid_road,lacks_protected_area,lacks_"
        "protected_pop_pct,lacks_research,lacks_gold,lacks_mana,lacks_gold_bars,lacks_building,lacks_food,"
        "promotion_remaining_ticks,no_progress_days\n", /* headers의 순서에 맞춰 "promotion_remaining_ticks,no_progress_days\n" 초기 데이터를 배치함 */
        "day,habitat_id,biome,target_count,actual_count,biomass_used,biomass_cap,hunted_12_days,predators,"
        "pressure_until,spawn_attempts_global,rejected_capacity_global,rejected_tiles_global,rejected_"
        "species_global\n", /* headers의 순서에 맞춰 "species_global\n" 초기 데이터를 배치함 */
        "day,kind,count,wild,livestock,injured_residents,deaths_total\n",
        "day,resource,buy_unit_cents,sell_unit_cents,base_buy_price,season_bp,event_bp,trade_pressure_bp,"
        "effective_bp,net_volume_today,price_clamped,stock,daily_remaining\n", /* headers의 순서에 맞춰 "effective_bp,net_volume_today,price_clamped,stock,daily_remaining\n" 초기 데이터를 배치함 */
        "day,warehouse_visits_total,manor_visits_total,path_cost_saved_estimate,travel_game_seconds,farm_"
        "worker_hours\n",
        "day,id,kind,owner,alive,age,hp,starve_days,x_milli,y_milli,threat_until_tick,attack_cooldown_" /* headers의 순서에 맞춰 "day,id,kind,owner,alive,age,hp,starve_days,x_milli,y_milli,threat_until_tick,attack… 초기 데이터를 배치함 */
        "milli\n",
        "day,id,type,workers,actual_minutes,effective_minutes,crop_eff_minutes,crop_carry,pending_harvest,"
        "service_credit,feed_milli,breed_cow,breed_pig,breed_sheep,breed_chicken\n", /* headers의 순서에 맞춰 "service_credit,feed_milli,breed_cow,breed_pig,breed_sheep,breed_chicken\n" 초기 데이터를 배치함 */
        "day,id,sex,appearance,job,state,at_target,inside,x_milli,y_milli,target_x,target_y,actual_minutes,"
        "efficiency_percent,health,hunger,mood,happiness,rest,water,safety,mission,shift,duty,leisure_day,"
        "education_day,workplace_serial\n", /* headers의 순서에 맞춰 "education_day,workplace_serial\n" 초기 데이터를 배치함 */
        "day,tick,raid_id,base_alive,summoned_alive,summons_total,deferred_summons,killed,escaped,gold_drop,"
        "mana_drop,food_drop,wood_drop,stone_drop,herbs_drop,logs_drop,clay_drop,bricks_drop,iron_ore_drop,"
        "coal_drop,iron_drop,gold_ore_drop,gold_bar_drop,leather_drop\n"}; /* headers의 순서에 맞춰 "coal_drop,iron_drop,gold_ore_drop,gold_bar_drop,leather_drop\n"} 초기 데이터를 배치함 */
    FILE **files[] = {&ctx->immigration, &ctx->promotion, &ctx->habitats,   &ctx->people,  &ctx->prices,
                      &ctx->hubs,        &ctx->animals,   &ctx->production, &ctx->workers, &ctx->raids};
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    for (int i = 0; i < 10; i++) {
        snprintf(path, sizeof(path), "%s/d%d_seed%d.%s.csv", out, difficulty, seed, names[i]);
        *files[i] = platform_fopen_utf8(path, "wb"); /* *files[i]: 한글 경로로 연 파일 스트림 저장 */
        if (!*files[i])
            return 0;
        fputs(headers[i], *files[i]); /* 문자열을 지정 스트림에 기록함 */
    }
    return 1; /* 1 반환 */
}
static void metric_close_details(MetricContext *ctx) { /* metric 닫기 details 관련 처리를 수행함 */
    FILE *files[] = {ctx->immigration, ctx->promotion, ctx->habitats,   ctx->people,  ctx->prices, /* *files[]: 배열·구조체 초기 항목을 지정함 */
                     ctx->hubs,        ctx->animals,   ctx->production, ctx->workers, ctx->raids};
    for (int i = 0; i < 10; i++)
        if (files[i]) /* files[i] 조건에 따라 분기함 */
            fclose(files[i]);
}
static void metric_details(MetricContext *ctx, const CoreSummaryView *s, const CoreImmigrationView *imm, /* metric_details 함수의 처리 범위를 정의함 */
                           const CoreExpansionRankView *rank) {
    const World *w = ctx->world;
    const ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int injured = 0, facility = 1, target = rank->target;
    if (ctx->immigration)
        fprintf(ctx->immigration, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", s->day, imm->last_day, /* 지정 스트림에 서식 문자열을 기록함 */
                exp_clamp(imm->next_day - s->day, 0, 3), imm->next_day, imm->reasons == 0, imm->reasons,
                imm->status, e->report_arrivals, e->report_arrival_type,
                s->permanent_population - e->report_arrivals + e->report_departures, s->permanent_population, /* exp_clamp 호출의 후속 인자를 지정함: s->permanent_population - e->report_arrivals + e->report_departures, … */
                imm->special_waves, imm->refill_day);
    CoreRankRequirementView conditions[24];
    int nc = core_expansion_rank_requirements(w, conditions, 24); /* nc: 초기값으로 core_expansion_rank_requirements 반환값 이용 */
    for (int c = 0; c < nc; c++)
        if (conditions[c].kind == 2 && !conditions[c].satisfied)
            facility = 0; /* facility: 0 저장 */
    if (ctx->promotion)
        fprintf(ctx->promotion, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", s->day, target,
                s->permanent_population < rank->population, s->average_happiness < rank->mood, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                s->valid_roads < rank->roads, s->protected_area < rank->area,
                s->protected_population * 100 < s->permanent_population * rank->protected_pct,
                s->research_done < rank->research, s->resources[CORE_RES_GOLD] < rank->gold, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                s->resources[CORE_RES_MANA] < rank->mana, s->resources[CORE_RES_GOLD_BAR] < rank->gold_bars,
                !facility,
                target == 1 && expansion_bank_have(w, CORE_RES_FOOD) < s->permanent_population * 8000, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                e->promotion_remaining, ctx->no_progress);
    for (int i = 0; i < e->region_count && ctx->habitats; i++) {
        const CoreHabitatView *r = &e->regions[i]; /* 생태 지역(r): 초기값으로 &e->regions[i] 이용 */
        int hunted = 0;
        for (int j = 0; j < 12; j++)
            hunted += e->region_hunt_days[i][j]; /* hunted: e->region_hunt_days[i][j] 더함 */
        fprintf(ctx->habitats, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", s->day, r->id, r->biome,
                r->target, r->count, r->biomass, r->capacity, hunted, r->aggressive, r->pressure_until,
                e->spawn_attempts, e->spawn_capacity_rejected, e->spawn_tile_rejected, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                e->spawn_species_rejected);
    }
    for (int i = 0; i < w->villager_count; i++) /* int i = 0부터 i < w->villager_count 동안 반복함 */
        injured += w->villagers[i]->health < 100;
    for (int kind = 0; kind < CORE_EXP_ANIMALS && ctx->people; kind++) {
        int wild = 0, livestock = 0; /* wild: 초기값으로 0, livestock = 0 이용 */
        for (int i = 0; i < e->animal_count; i++)
            if (e->animals[i].alive && e->animals[i].kind == kind) {
                wild += !e->animals[i].owner; /* wild: !e->animals[i].owner 더함 */
                livestock += e->animals[i].owner != 0;
            }
        fprintf(ctx->people, "%d,%d,%d,%d,%d,%d,%d\n", s->day, kind, wild + livestock, wild, livestock, /* 지정 스트림에 서식 문자열을 기록함 */
                injured, w->stats.villagers_died);
    }
    if (ctx->prices) { /* ctx->prices 조건에 따라 분기함 */
        CoreMarketView market;
        core_get_market(w, &market);
        for (int r = 1; r < 15; r++) { /* int r = 1부터 r < 15 동안 반복함 */
            CoreTradeQuote buy, sell;
            core_expansion_quote(w, r, 1, &buy);
            core_expansion_quote(w, r, -1, &sell); /* 배치·건설에 필요한 실제 자원과 거부 원인을 조회함 */
            fprintf(ctx->prices, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", s->day, r, buy.unit_cents,
                    sell.unit_cents, market.base_price[r], buy.season_bp, buy.event_bp, buy.pressure_bp,
                    buy.rate_bp, e->trade_volume[r], /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                    buy.rate_bp != buy.season_bp + buy.event_bp + buy.pressure_bp, buy.stock, buy.remaining); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        }
    }
    if (ctx->hubs) /* ctx->hubs 조건에 따라 분기함 */
        fprintf(ctx->hubs, "%d,%d,%d,%d,%.2f,%.2f\n", s->day, e->hub_visits, e->manor_visits,
                e->saved_travel_ticks, e->last_travel_minutes * 60.0, e->last_farm_minutes / 60.0); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
}
/* 퇴근 직전의 실제 근무 누적과 개체 상태를 별도로 남깁니다. */
static void metric_work_details(MetricContext *ctx) { /* metric 작업 details 관련 처리를 수행함 */
    const World *w = ctx->world;
    const ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int day = exp_day(w);
    for (int i = 0; i < e->animal_count && ctx->animals; i++) {
        const CoreAnimalView *a = &e->animals[i]; /* 동물(a): 초기값으로 &e->animals[i] 이용 */
        if (!a->owner && !expansion_is_phantom(a->kind))
            continue;
        fprintf(ctx->animals, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", day, a->id, a->kind, a->owner, /* 지정 스트림에 서식 문자열을 기록함 */
                a->alive, a->age, a->hp, a->starve_days, a->x_milli, a->y_milli, a->threat_until_tick,
                a->attack_cooldown_milli); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    }
    for (int i = 0; i < w->building_count && ctx->production; i++) {
        const Building *b = w->buildings[i]; /* 건물(b): 초기값으로 w->buildings[i] 이용 */
        if (expansion_spec(b->type)->flags & (CORE_EXP_WALL | CORE_EXP_GATE))
            continue;
        fprintf(ctx->production, "%d,%d,%d,%d,%.3f,%.3f,%.3f,%d,%d,%d,%d,%d,%d,%d,%d\n", day, b->id, b->type, /* 지정 스트림에 서식 문자열을 기록함 */
                b->worker_count, b->actual_work_milli / 1000.0, b->daily_work_milli / 1000.0,
                b->crop_labor_milli / 1000.0, b->crop_work_carry, b->pending_harvest_milli,
                b->service_credit_milli, b->feed_milli, b->breeding_progress[0], b->breeding_progress[1], /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                b->breeding_progress[2], b->breeding_progress[3]);
    }
    for (int i = 0; i < w->villager_count && ctx->workers; i++) { /* int i = 0부터 i < w->villager_count && ctx->workers 동안 반복함 */
        const Villager *v = w->villagers[i];
        int job = v->workplace ? v->workplace->type : -1;
        fprintf(ctx->workers, /* 지정 스트림에 서식 문자열을 기록함 */
                "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", day,
                v->id, v->sex, v->appearance, job, v->state, v->at_target, v->inside_building,
                v->current_x_milli, v->current_y_milli, v->target_x, v->target_y, v->work_day_minutes, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                job >= 0 ? expansion_work_percent(w, v, job) : 0, v->health, v->needs.hunger, v->mood,
                v->happiness, v->needs.rest, v->water, v->needs.safety, v->mission, v->shift_kind,
                v->duty_minutes, v->leisure_day, v->education_day, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                v->workplace ? v->workplace->type_serial : 0); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    }
}
static void metric_raid_details(MetricContext *ctx) { /* metric 습격 details 관련 처리를 수행함 */
    if (!ctx->raids)
        return;
    const World *w = ctx->world; /* 월드(w): 초기값으로 ctx의 월드(world) 이용 */
    const Raid *r = &w->threat.raid;
    int base = 0, summoned = 0;
    for (int i = 0; i < r->enemy_count; i++) /* int i = 0부터 i < r->enemy_count 동안 반복함 */
        if (r->enemies[i].state == CORE_ENEMY_ALIVE) {
            base += !r->enemies[i].summoner_id;
            summoned += r->enemies[i].summoner_id != 0; /* summoned: r->enemies[i].summoner_id != 0 더함 */
        }
    fprintf(ctx->raids, "%d,%d,%d,%d,%d,%d,%d,%d,%d", exp_day(w), w->clock.tick, r->id, base, summoned,
            w->expansion->summons_total, w->expansion->deferred_summons, r->killed, r->escaped); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    for (int i = 0; i < 15; i++)
        fprintf(ctx->raids, ",%d", w->expansion->raid_drops[i]);
    fputc('\n', ctx->raids); /* 문자 하나를 파일 스트림에 기록함 */
}
static void metric_header(FILE *f) { /* metric_header 함수의 처리 범위를 정의함 */
    fputs( /* 문자열을 지정 스트림에 기록함 */
        "seed,difficulty,day,year,season,rank,promotion_state,permanent_pop,contract_pop,immigration_arrived,"
        "immigration_type,voluntary_departures,voluntary_departures_blocked_floor8,deaths,avg_happiness,avg_"
        "mood,food,gold,wood,coal,livestock_count,wild_count,wild_biomass_total,habitat_regions,habitat_" /* 파일 스트림(files)의 순서에 맞춰 "mood,food,gold,wood,coal,livestock_count,wild_count,wild_biomass_total,habitat_regi… 초기 데이터를 배치함 */
        "overcapacity,active_water_bodies,valid_roads,protected_area,protected_pop_pct,completed_research,"
        "idle_travel_seconds,warehouse_hub_visits,manor_hub_visits,market_price_food,market_price_iron,"
        "market_volume_food,raid_active,sim_ms,render_ms,outcome,population,logs,stone,farm_worker_hours," /* 파일 스트림(files)의 순서에 맞춰 "market_volume_food,raid_active,sim_ms,render_ms,outcome,population,logs,stone,farm_… 초기 데이터를 배치함 */
        "arrivals_block_reason,housing_free,water_coverage,food_days,heal_treated,healing_herbs_used,clinic_"
        "treated,fisher_food,lake_quota,hunted_today,predicted_event_total,false_prediction_count,merchant_"
        "visit_id,merchant_offers,traded_recipe_id,harvest_total,harvest_released,harvest_deferred,cash_" /* 파일 스트림(files)의 순서에 맞춰 "visit_id,merchant_offers,traded_recipe_id,harvest_total,harvest_released,harvest_de… 초기 데이터를 배치함 */
        "balance,frame_p95_ms\n",
        f); /* fputs 호출의 후속 인자를 지정함: f) */
}
static void metric_event(void *context, const CoreEventView *event) { /* metric 사건 관련 처리를 수행함 */
    MetricContext *ctx = (MetricContext *)context; /* ctx: 초기값으로 (MetricContext *)context 이용 */
    CoreImmigrationView imm;
    CoreExpansionRankView rank;
    CoreTradeQuote quote; /* quote 저장 공간을 선언함 */
    if (!ctx->events)
        return;
    CoreSummaryView s; /* 월드 요약(s) 저장 공간을 선언함 */
    core_get_summary(ctx->world, &s);
    if (event->type == -1 && ctx->day != s.day) {
        ctx->no_progress = /* if의 조건식에 ctx->no_progress = 항목을 결합함 */
            s.permanent_population > ctx->pop || s.rank > ctx->rank || s.research_done > ctx->research
                ? 0
                : ctx->no_progress + 1; /* ctx->no_progress의 초기값·계산식을 이어 구성함 */
        ctx->day = s.day;
        ctx->pop = s.permanent_population;
        ctx->rank = s.rank; /* ctx의 등급(rank): s의 등급(rank) 저장 */
        ctx->research = s.research_done;
    }
    core_expansion_immigration(ctx->world, &imm); /* 이주 처리에 core_expansion_immigration 함수를 이용함 */
    core_expansion_rank(ctx->world, &rank);
    core_expansion_quote(ctx->world, CORE_RES_FOOD, 1, &quote);
    if (event->type == -1) /* event->type == -1 조건에 따라 분기함 */
        metric_details(ctx, &s, &imm, &rank);
    if (event->type == -1 || event->type == CORE_EVT_RAID_STARTED || event->type == CORE_EVT_RAID_ENDED ||
        event->type == CORE_EVT_ENEMY_KILLED) /* if의 조건식에 event->type == CORE_EVT_ENEMY_KILLED) 항목을 결합함 */
        metric_raid_details(ctx);
    fprintf(ctx->events, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            exp_day(ctx->world), ctx->world->clock.tick, event->type, event->a, event->b, event->c, /* 현재 틱에서 1부터 시작하는 일자를 계산함 */
            imm.reasons, imm.status, rank.reason, ctx->world->expansion->arrived_today,
            ctx->world->expansion->hub_visits, ctx->world->expansion->manor_visits,
            ctx->world->expansion->saved_travel_ticks, quote.rate_bp, quote.pressure_bp, ctx->no_progress, /* exp_day 호출의 후속 인자를 지정함: ctx->world->expansion->saved_travel_ticks, quote.rate_bp, quote.press… */
            ctx->world->expansion->spawn_attempts, ctx->world->expansion->spawn_capacity_rejected,
            ctx->world->expansion->spawn_tile_rejected, ctx->world->expansion->spawn_species_rejected,
            event->cause_kind, event->source_id, event->source_type, event->event_tick); /* exp_day 호출의 후속 인자를 지정함: event->cause_kind, event->source_id, event->source_type, event->event… */
}
static void metric_row(FILE *f, const World *w, double sim_ms) { /* metric 행 관련 처리를 수행함 */
    CoreSummaryView s; /* 월드 요약(s) 저장 공간을 선언함 */
    CoreTradeQuote food, iron;
    const ExpansionState *e = w->expansion;
    int livestock = 0; /* 가축(livestock): 초기값으로 0 이용 */
    double travel = e->last_travel_minutes * 60.0, farm = e->last_farm_minutes / 60.0;
    core_get_summary(w, &s);
    core_expansion_quote(w, CORE_RES_FOOD, 1, &food); /* 배치·건설에 필요한 실제 자원과 거부 원인을 조회함 */
    core_expansion_quote(w, CORE_RES_IRON, 1, &iron);
    for (int i = 0; i < e->animal_count; i++)
        livestock += e->animals[i].alive && e->animals[i].owner; /* 가축(livestock): e->animals[i].alive && e->animals[i].owner 더함 */
    fprintf(f,
            "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.2f,%"
            "d,%d,%.2f,%.2f,%d,%d,%.3f,,%d,%d,%d,%d,%.2f", /* 파일 스트림(files)의 순서에 맞춰 "d,%d,%.2f,%.2f,%d,%d,%.3f,,%d,%d,%d,%d,%.2f" 초기 데이터를 배치함 */
            s.seed, s.difficulty, s.day, s.year, s.season, s.rank, s.promotion_state, s.permanent_population,
            s.contractors, e->report_arrivals, e->report_arrival_type, e->report_departures, e->report_floor8,
            e->report_deaths, s.average_happiness, s.average_mood, s.resources[CORE_RES_FOOD], /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            s.resources[CORE_RES_GOLD], s.resources[CORE_RES_WOOD], s.resources[CORE_RES_COAL], livestock,
            s.wild_count, s.wild_biomass, s.habitat_regions, s.habitat_overcapacity, e->water_count,
            s.valid_roads, s.protected_area, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            s.permanent_population ? s.protected_population * 100 / s.permanent_population : 0,
            s.research_done, travel, s.warehouse_hub_visits, s.manor_hub_visits, food.unit_cents / 100.0,
            iron.unit_cents / 100.0, e->trade_volume[CORE_RES_FOOD], s.raid_id != 0, sim_ms, s.outcome, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            s.population, s.resources[CORE_RES_LOGS], s.resources[CORE_RES_STONE], farm);
    CoreImmigrationView immigration;
    core_expansion_immigration(w, &immigration); /* 이주 처리에 core_expansion_immigration 함수를 이용함 */
    int treated = 0, clinic = 0, predictions = 0, false_predictions = 0, hunted = 0;
    int64_t total = 0, released = 0, deferred = 0, quota = 0;
    for (int i = 0; i < w->building_count; i++) { /* int i = 0부터 i < w->building_count 동안 반복함 */
        const Building *b = w->buildings[i];
        if (expansion_is_medical(b->type)) {
            treated += b->visits_today; /* treated: b의 visits_today 더함 */
            if (b->type == CORE_BLD_CLINIC)
                clinic += b->visits_today; /* clinic: b의 visits_today 더함 */
        }
        if (expansion_spec(b->type)->annual_yield) {
            total += b->annual_harvest_total; /* 합계(total): b의 annual 수확 전체(annual_harvest_total) 더함 */
            released += b->annual_harvest_released;
            deferred += expansion_harvest_deferred(b) + b->pending_harvest_milli; /* deferred: expansion_harvest_deferred(b) + b->pending_harvest_milli 더함 */
        }
        predictions += b->forecast_count;
        for (int j = 0; j < b->forecast_count; j++) /* int j = 0부터 j < b->forecast_count 동안 반복함 */
            false_predictions += !b->forecast_meta[j][1];
    }
    for (int i = 0; i < e->region_count; i++) /* int i = 0부터 i < e->region_count 동안 반복함 */
        hunted += e->region_hunt_days[i][s.day % 12];
    for (int i = 1; i <= e->water_count; i++) {
        CoreWaterView water; /* 물(water) 저장 공간을 선언함 */
        if (core_expansion_water(w, i, &water) == CORE_OK)
            quota += water.capacity_milli; /* quota: water의 용량 천분단위(capacity_milli) 더함 */
    }
    fprintf(f, ",%d,%d,%.3f,%.3f,%d,%d,%d,,%lld,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%.3f,%d,\n", immigration.reasons,
            immigration.vacant, s.permanent_population ? s.water_served / (double)s.permanent_population : 0, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            s.permanent_population ? s.resources[CORE_RES_FOOD] / (double)s.permanent_population : 0, treated,
            -w->ledger.today[CORE_RES_HERBS][CORE_LEDGER_HEALING], clinic, (long long)quota, hunted,
            predictions, false_predictions, e->wandering.visit_id, e->wandering.offer_count, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            e->wandering.last_offer, total / 1000.0, released / 1000.0, deferred / 1000.0,
            s.resources[CORE_RES_GOLD]); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
}
#endif
