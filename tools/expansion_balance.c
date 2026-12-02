/* expansion_balance.c — 확장 저장 진단과 실제 C 이동을 포함한 장기 경제 검사 */
#include "expansion_metrics.h"
#include "fortification_plan.h"
#include "platform.h" /* platform.h의 선언을 이용함 */
#include "session.h"
#include "sim.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */
#include <time.h>

static void print_summary(CoreWorld *world) { /* print 요약 관련 처리를 수행함 */
    CoreSummaryView s; /* 월드 요약(s) 저장 공간을 선언함 */
    CoreExpansionRankView rank;
    CoreBuildingView buildings[4096];
    CoreVillagerView villagers[512]; /* villagers[512] 저장 공간을 선언함 */
    int32_t n = 0;
    int i;
    (void)core_get_summary(world, &s); /* 월드 요약을 출력 구조체로 읽음 */
    (void)core_expansion_rank(world, &rank);
    printf("day=%d pop=%d permanent=%d mood=%d rank=%d roads=%d area=%d protected=%d housing=%d water=%d "
           "outcome=%d next_reason=%d\n", /* "outcome: %d next_reason=%d\n" 저장 */
           s.day, s.population, s.permanent_population, s.average_happiness, s.rank, s.valid_roads,
           s.protected_area, s.protected_population, s.housing_capacity, s.water_served, s.outcome,
           rank.reason); /* "outcome의 초기값·계산식을 이어 구성함 */
    CoreDragonRaidView dragon;
    core_get_dragon_raid(world,&dragon,sizeof(dragon));
    int air=0,claims=0; /* 공중(air): 초기값으로 0,claims=0 이용 */
    for(int j=0;j<world->building_count;j++) {
        Building *b=world->buildings[j];
        air+=b->state==CORE_BSTATE_ACTIVE && core_building_can_hit_air(b->type) && expansion_working_count(world,b)>0; /* 공중(air): b->state==CORE_BSTATE_ACTIVE && core_building_can_hit_air(b->type) && exp… 더함 */
    }
    for(int j=0;j<CORE_ACHIEVEMENT_COUNT;j++)claims+=world->achievements.claimed[j]!=0;
    printf("BATTLE_TIME,%d,%d,%d,%d,%d,%d,%d\n",dragon.elapsed_milli,dragon.spawn_direction,dragon.spawn_tick,s.keep_x,s.keep_y,s.map_width,s.map_height); /* 콘솔에 서식 문자열을 출력함 */
    int settled=0,net_gold=0;
    for(int j=0;j<CORE_RAID_HISTORY;j++) {
        const CoreRaidResultView *report=&world->battle.saved.history[j]; /* 보고서(report): 초기값으로 &world->battle.saved.history[j] 이용 */
        if(report->raid_id){settled++;net_gold+=report->loot[CORE_RES_GOLD]+report->bonus[CORE_RES_GOLD]-report->stolen[CORE_RES_GOLD];}
    }
    printf("BATTLE_RAID,%d,%d\n",settled,net_gold); /* 콘솔에 서식 문자열을 출력함 */
    printf("BATTLE,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",s.day,s.rank,world_keep(world)->hp,world_keep_max_hp(s.rank),dragon.state,dragon.hp,dragon.max_hp,dragon.phase,world->battle.saved.wyvern_kills,air,claims,world->battle.saved.victory_recorded);
    printf("nature=%d disaster_day=%d alarm=%d\n", world->nature.event, world->expansion->disaster_day,
           world->expansion->alarm); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    for (i = 0; i < 15; i++)
        printf("%s=%d (%+d) ", core_expansion_resource_key(i), s.resources[i], s.resource_delta[i]);
    puts(""); /* 문자열과 줄바꿈을 콘솔에 출력함 */
    (void)core_copy_buildings(world, buildings, 4096, &n);
    for (i = 0; i < n; i++)
        printf( /* 콘솔에 서식 문자열을 출력함 */
            "b=%d type=%d x=%d y=%d worker=%d/%d active=%d labor=%d pending=%d door=%d,%d road=%d "
            "connected=%d\n",
            buildings[i].id, buildings[i].type, buildings[i].x, buildings[i].y, buildings[i].workers, /* "connected의 초기값·계산식을 이어 구성함 */
            buildings[i].worker_slots, buildings[i].state, buildings[i].crop_labor_milli,
            buildings[i].pending_harvest_milli, buildings[i].door_x, buildings[i].door_y,
            world->grid.road[grid_index(&world->grid, buildings[i].door_x, buildings[i].door_y)], /* "connected의 초기값·계산식을 이어 구성함 */
            world->expansion->connected[grid_index(&world->grid, buildings[i].door_x, buildings[i].door_y)]);
    (void)core_copy_villagers(world, villagers, 512, &n);
    for (i = 0; i < n; i++) /* i = 0부터 i < n 동안 반복함 */
        printf("v=%d mood=%d health=%d hunger=%d home=%d job=%d state=%d at=%d inside=%d target=%d,%d\n",
               villagers[i].id, villagers[i].mood, villagers[i].health, villagers[i].hunger,
               villagers[i].home_id, villagers[i].job, villagers[i].state, villagers[i].at_target, /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
               villagers[i].inside_building, villagers[i].target_x, villagers[i].target_y);
    {
        uint8_t *terrain = (uint8_t *)calloc((size_t)s.map_width * s.map_height, 1); /* 지형(terrain): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
        BotFortificationPlan plan;
        int r, x, y;
        (void)core_copy_buildings(world, buildings, 4096, &n); /* 건물목록 처리를 복사함 (core_copy_buildings) */
        if (terrain && core_copy_terrain(world, terrain, s.map_width * s.map_height) == CORE_OK &&
            bot_fortification_plan(terrain, s.map_width, s.map_height, s.keep_x, s.keep_y, &plan))
            for (r = 0; r < 4; r++) /* r = 0부터 r < 4 동안 반복함 */
                if (plan.valid[r]) {
                    printf("ring=%d bounds=%d,%d..%d,%d\n", r, plan.bounds[r][0], plan.bounds[r][1],
                           plan.bounds[r][2], plan.bounds[r][3]); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
                    for (y = plan.bounds[r][1]; y <= plan.bounds[r][3]; y++)
                        for (x = plan.bounds[r][0]; x <= plan.bounds[r][2]; x++)
                            if (bot_fortification_boundary(&plan, x, y, r)) { /* bot_fortification_boundary(&plan, x, y, r) 조건에 따라 분기함 */
                                int b, found = 0;
                                for (b = 0; b < n; b++)
                                    if (x >= buildings[b].x && y >= buildings[b].y && /* x >= buildings[b].x && y >= buildings[b].y && 조건에 따라 분기함 */
                                        x < buildings[b].x + buildings[b].w &&
                                        y < buildings[b].y + buildings[b].h) {
                                        if (!(buildings[b].kind_flags & (CORE_EXP_WALL | CORE_EXP_GATE)) || /* !(buildings[b].kind_flags & (CORE_EXP_WALL | CORE_EXP_GATE)) || 조건에 따라 분기함 */
                                            buildings[b].state != CORE_BSTATE_ACTIVE)
                                            printf("boundary=%d,%d owner=%d type=%d state=%d\n", x, y,
                                                   buildings[b].id, buildings[b].type, buildings[b].state); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
                                        found = 1;
                                        break; /* 현재 반복 또는 선택 분기를 종료함 */
                                    }
                                if (!found && !r) {
                                    CorePlacementView p; /* p 저장 공간을 선언함 */
                                    (void)core_can_place_rotated(world, CORE_BLD_PALISADE, x, y, 0, &p);
                                    printf("missing=%d,%d reason=%d\n", x, y, p.result); /* 콘솔에 서식 문자열을 출력함 */
                                }
                            }
                } /* 현재 조건·반복 블록의 처리를 마침 */
        free(terrain); /* 지형(terrain)의 동적 메모리를 해제함 */
    }
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args;
    int days = 200, seeds = 48, first_seed = 1, only_difficulty = -1, i, d, failures = 0;
    int require_protection_by = 0, unqualified = 0; /* require 보호구역 by(require_protection_by): 초기값으로 0, unqualified = 0 이용 */
    const char *data = "game/data", *out = "build/reports/balance/detailed";
    if (!game_arguments(&args, argc, argv))
        return 2; /* 2 반환 */
    for (i = 1; i < args.count; i++) {
        const char *key = args.values[i];
        if (i + 1 >= args.count) { /* i + 1 >= args.count 조건에 따라 분기함 */
            game_arguments_free(&args);
            return 2; /* 2 반환 */
        }
        if (!strcmp(key, "--inspect")) {
            CoreWorld *world = NULL; /* 월드(world): 초기값으로 널 포인터 이용 */
            int32_t line = 0;
            int rc = core_load(args.values[++i], NULL, &world, &line);
            printf("load=%d line=%d\n", rc, line); /* 콘솔에 서식 문자열을 출력함 */
            if (world) {
                print_summary(world);
                core_destroy(world); /* 월드와 소유 메모리를 해제함 */
            }
            game_arguments_free(&args);
            return rc == CORE_OK ? 0 : 1; /* rc == CORE_OK ? 0 : 1 반환 */
        } else if (!strcmp(key, "--days"))
            days = atoi(args.values[++i]);
        else if (!strcmp(key, "--seeds")) /* 앞 조건이 아니면 !strcmp(key, "--seeds") 조건에 따라 분기함 */
            seeds = atoi(args.values[++i]);
        else if (!strcmp(key, "--seed"))
            first_seed = atoi(args.values[++i]); /* 첫값 시드(first_seed): atoi 반환값 저장 */
        else if (!strcmp(key, "--difficulty"))
            only_difficulty = atoi(args.values[++i]);
        else if (!strcmp(key, "--require-protection-by")) /* 앞 조건이 아니면 !strcmp(key, "--require-protection-by") 조건에 따라 분기함 */
            require_protection_by = atoi(args.values[++i]);
        else if (!strcmp(key, "--data"))
            data = args.values[++i]; /* 데이터(data): args.values[++i] 저장 */
        else if (!strcmp(key, "--out"))
            out = args.values[++i];
        else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            game_arguments_free(&args);
            return 2; /* 2 반환 */
        }
    }
    if (days < 1 || days > 1000 || seeds < 1 || seeds > 512 || first_seed < 0 || only_difficulty < -1 || /* days < 1 || days > 1000 || seeds < 1 || seeds > 512 || first_seed < 0 || only_difficulty < -1 || 조건에 따라 분기함 */
        only_difficulty > 2 || require_protection_by < 0 || require_protection_by > days) {
        game_arguments_free(&args);
        return 2; /* 2 반환 */
    }
    if (!game_make_dirs(out)) {
        game_arguments_free(&args); /* 해석한 실행 인자용 메모리를 해제함 */
        return 1;
    }
    for (d = 0; d < 3; d++) /* d = 0부터 d < 3 동안 반복함 */
        if (only_difficulty < 0 || d == only_difficulty)
            for (i = 0; i < seeds; i++) {
                GameSession *s = (GameSession *)calloc(1, sizeof(*s)); /* 게임 세션(s): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
                char path[GAME_PATH_BYTES], save[GAME_PATH_BYTES];
                FILE *csv, *eventcsv;
                MetricContext context = {0}; /* 문맥(context): 모든 필드를 0으로 초기화함 */
                int logged_day = 0, work_logged_day = 0;
                clock_t metric_started = clock();
                int tick, last_day = 0, rc, first_protection = 0, peak_area = 0, peak_protected = 0; /* int tick, last_day: 0, rc, first_protection = 0, peak_area = 0, peak_protected = 0 저장 */
                uint64_t before = 0, after = 0;
                if (!s) {
                    failures++; /* failures를 1 증가시킴 */
                    continue;
                }
                rc = game_session_init(s, data); /* rc: game_session_init 반환값 저장 */
                s->ruleset = 1;
                if (rc == CORE_OK)
                    rc = game_session_new(s, u8"확장 밸런스", first_seed + i, d); /* rc: 새 게임 세션 생성 결과 저장 */
                (void)snprintf(path, sizeof(path), "%s/d%d_seed%d.csv", out, d, first_seed + i);
                csv = platform_fopen_utf8(path, "wb");
                if (!csv || rc != CORE_OK) { /* !csv || rc != CORE_OK 조건에 따라 분기함 */
                    if (csv)
                        fclose(csv);
                    game_session_free(s); /* 세션 소유 객체와 월드를 해제함 */
                    free(s);
                    failures++;
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                }
                snprintf(path, sizeof(path), "%s/d%d_seed%d.events.csv", out, d, first_seed + i);
                eventcsv = platform_fopen_utf8(path, "wb"); /* eventcsv: 한글 경로로 연 파일 스트림 저장 */
                context.events = eventcsv;
                context.world = s->world;
                if (!metric_open_details(&context, out, d, first_seed + i)) /* !metric_open_details(&context, out, d, first_seed + i) 조건에 따라 분기함 */
                    failures++;
                s->on_event = metric_event;
                s->event_context = &context; /* s의 사건 문맥(event_context): 문맥(context) 저장 */
                if (eventcsv)
                    fputs("day,tick,event,entity,a,b,immigration_reasons,immigration_status,promotion_reason,"
                          "arrivals,hub_visits,manor_visits,saved_travel_ticks,food_rate_bp,food_pressure_bp," /* 순서에 맞춰 "arrivals,hub_visits,manor_visits,saved_travel_ticks,food_rate_bp,food_pressure_bp," 초기 데이터를 배치함 */
                          "no_progress_n_days,spawn_attempts,spawn_capacity_rejected,spawn_tile_rejected,"
                          "spawn_species_rejected,cause_kind,source_id,source_type,event_tick\n",
                          eventcsv); /* fputs 호출의 후속 인자를 지정함: eventcsv) */
                else
                    failures++;
                metric_header(csv); /* metric_header 함수를 호출함 */
                for (tick = 0; tick < days * 144 && s->summary.outcome != CORE_OUTCOME_LOST; tick++) {
                    if (last_day != s->summary.day) {
                        CoreSummaryView *p = &s->summary; /* 월드 요약(p): 초기값으로 &s의 요약(summary) 이용 */
                        if (core_validate(s->world) != 0) {
                            fprintf(stderr, "validate failed: difficulty=%d seed=%d day=%d violations=%d\n",
                                    d, first_seed + i, p->day, core_validate(s->world)); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                            failures++;
                            break; /* 현재 반복 또는 선택 분기를 종료함 */
                        }
                        last_day = p->day;
                        if (p->protected_area > peak_area) /* p->protected_area > peak_area 조건에 따라 분기함 */
                            peak_area = p->protected_area;
                        if (p->protected_population > peak_protected)
                            peak_protected = p->protected_population; /* peak 보호구역(peak_protected): p의 보호구역 개체수(protected_population) 저장 */
                        if (!first_protection && p->protected_area >= 25 && p->protected_population > 0)
                            first_protection = p->day;
                        if (sim_expansion_bot_daily(s->world) != CORE_OK) { /* sim_expansion_bot_daily(s->world) != CORE_OK 조건에 따라 분기함 */
                            fprintf(stderr, "bot failed: difficulty=%d seed=%d day=%d\n", d, first_seed + i,
                                    p->day);
                            failures++; /* failures를 1 증가시킴 */
                            break; /* 현재 반복 또는 선택 분기를 종료함 */
                        }
                    }
                    if (s->summary.minute_of_day == 720) /* s->summary.minute_of_day == 720 조건에 따라 분기함 */
                        sim_expansion_bot_trade(s->world);
                    rc = game_session_step(s, 10);
                    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
                        fprintf(stderr, "step failed: difficulty=%d seed=%d day=%d result=%d\n", d,
                                first_seed + i, s->summary.day, rc);
                        failures++; /* failures를 1 증가시킴 */
                        break;
                    }
                    if (s->summary.minute_of_day >= 360 && logged_day != s->summary.day) { /* s->summary.minute_of_day >= 360 && logged_day != s->summary.day 조건에 따라 분기함 */
                        clock_t now = clock();
                        metric_row(csv, s->world, (now - metric_started) * 1000.0 / CLOCKS_PER_SEC);
                        metric_started = now; /* metric_started: now 저장 */
                        logged_day = s->summary.day;
                        CoreEventView checkpoint = {0};
                        checkpoint.type = -1; /* checkpoint의 종류(type): -1 저장 */
                        metric_event(&context, &checkpoint);
                    }
                    if (s->summary.minute_of_day >= 1430 && work_logged_day != s->summary.day) { /* s->summary.minute_of_day >= 1430 && work_logged_day != s->summary.day 조건에 따라 분기함 */
                        metric_work_details(&context);
                        work_logged_day = s->summary.day; /* 작업 logged 일(work_logged_day): s->summary.day 저장 */
                    }
                    /* 하루 중 충족한 장기 행복도와 보호구역 조건으로 승급합니다. */
                    if (s->summary.rank_ready) {
                        int32_t why = 0;
                        if (core_rank_up(s->world, &why) == CORE_OK && game_session_refresh(s) != CORE_OK) { /* core_rank_up(s->world, &why) == CORE_OK && game_session_refresh(s) != CORE_OK 조건에 따라 분기함 */
                            failures++;
                            break; /* 현재 반복 또는 선택 분기를 종료함 */
                        }
                    }
                } /* 현재 조건·반복 블록의 처리를 마침 */
                fclose(csv);
                if (eventcsv)
                    fclose(eventcsv); /* 파일 스트림을 닫음 */
                metric_close_details(&context);
                s->on_event = NULL;
                s->event_context = NULL; /* s의 사건 문맥(event_context): 널 포인터 저장 */
                (void)snprintf(save, sizeof(save), "%s/d%d_seed%d.sav", out, d, first_seed + i);
                {
                    int hash_result = core_state_hash(s->world, &before); /* 해시 결과(hash_result): 초기값으로 core_state_hash 반환값 이용 */
                    int save_result = hash_result == CORE_OK ? core_save(s->world, save) : hash_result;
                    int load_result = save_result == CORE_OK ? game_session_load(s, save, NULL) : save_result;
                    int after_result = /* int hash_result의 초기값·계산식을 이어 구성함 */
                        load_result == CORE_OK ? core_state_hash(s->world, &after) : load_result;
                    if (hash_result != CORE_OK || save_result != CORE_OK || load_result != CORE_OK ||
                        after_result != CORE_OK || before != after) { /* if의 조건식에 after_result != CORE_OK || before != after) { 항목을 결합함 */
                        fprintf(stderr,
                                "save roundtrip failed: difficulty=%d seed=%d day=%d hash=%d save=%d load=%d "
                                "after=%d before=%llu after_hash=%llu validate=%d\n", /* "after: %d before=%llu after_hash=%llu validate=%d\n" 저장 */
                                d, first_seed + i, s->summary.day, hash_result, save_result, load_result,
                                after_result, (unsigned long long)before, (unsigned long long)after,
                                core_validate(s->world)); /* 월드의 불변 조건을 검사하고 위반 개수를 반환함 */
                        failures++;
                        if (load_result == CORE_OK) {
                            char diagnostic[GAME_PATH_BYTES]; /* diagnostic[GAME_PATH_BYTES] 저장 공간을 선언함 */
                            (void)snprintf(diagnostic, sizeof(diagnostic), "%s/d%d_seed%d.reloaded.sav", out,
                                           d, first_seed + i);
                            (void)core_save(s->world, diagnostic); /* 현재 월드를 검사합과 함께 원자적으로 저장함 */
                        }
                    }
                } /* 현재 조건·반복 블록의 처리를 마침 */
                if (require_protection_by && (!first_protection || first_protection > require_protection_by))
                    unqualified++;
                printf("difficulty=%d seed=%d day=%d pop=%d rank=%d outcome=%d first_protection=%d " /* 콘솔에 서식 문자열을 출력함 */
                       "peak_area=%d peak_protected=%d qualified=%d errors=%d save_skipped=%d hash_match=%d "
                       "hash=%llu\n",
                       d, first_seed + i, s->summary.day, s->summary.population, s->summary.rank, /* "hash의 초기값·계산식을 이어 구성함 */
                       s->summary.outcome, first_protection, peak_area, peak_protected,
                       first_protection > 0 &&
                           (!require_protection_by || first_protection <= require_protection_by), /* "hash의 초기값·계산식을 이어 구성함 */
                       failures, 0, before != 0 && before == after, (unsigned long long)after);
                fflush(stdout);
                game_session_free(s); /* 세션 소유 객체와 월드를 해제함 */
                free(s);
            }
    game_arguments_free(&args); /* 해석한 실행 인자용 메모리를 해제함 */
    return failures || unqualified ? 1 : 0;
}
