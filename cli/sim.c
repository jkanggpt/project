/* sim.c — 공용 실행기를 사용하는 콘솔 시뮬레이션과 불변 조건 검사 */
#include "sim.h"
#include "format.h"
#include "platform.h" /* platform.h의 선언을 이용함 */
#include "session.h"
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>
#include <time.h>

typedef struct BotContext { /* BotContext 구조체의 멤버 구성을 정의함 */
    CoreWorld *world;
    CoreSummaryView summary;
    CoreBuildingView *buildings; /* 동적 배열 */
    int32_t building_count;
    int32_t building_capacity;
    int32_t keep_door_x; /* 영주관 door 가로좌표(keep_door_x) 저장 공간을 선언함 */
    int32_t keep_door_y;
} BotContext;

static int refresh_buildings(BotContext *bot) { /* 건물목록 처리를 갱신함 */
    int32_t rc;
    (void)core_get_summary(bot->world, &bot->summary);
    rc = core_copy_buildings(bot->world, bot->buildings, bot->building_capacity, &bot->building_count); /* rc: core_copy_buildings 반환값 저장 */
    if (rc == CORE_ERR_BUFFER_TOO_SMALL) {
        int32_t capacity = bot->building_count + 32;
        CoreBuildingView *grown = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            (CoreBuildingView *)realloc(bot->buildings, (size_t)capacity * sizeof(CoreBuildingView));
        if (grown == NULL) {
            return 0; /* 0 반환 */
        }
        bot->buildings = grown;
        bot->building_capacity = capacity; /* bot의 건물 용량(building_capacity): 용량(capacity) 저장 */
        rc = core_copy_buildings(bot->world, bot->buildings, bot->building_capacity, &bot->building_count);
    }
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        return 0;
    }
    bot->keep_door_x = bot->summary.keep_x; /* bot의 영주관 door 가로좌표(keep_door_x): bot->summary.keep_x 저장 */
    bot->keep_door_y = bot->summary.keep_y + 2;
    return 1; /* 1 반환 */
}

static void write_csv_row(FILE *out, const CoreSummaryView *summary) { /* csv 행 처리를 기록함 */
    int i; /* i 저장 공간을 선언함 */
    fprintf(out, "%d,%d,%d", (int)summary->day, (int)summary->year, (int)summary->season);
    for (i = 0; i < CORE_RES_COUNT; i++) {
        fprintf(out, ",%d", (int)summary->resources[i]); /* 지정 스트림에 서식 문자열을 기록함 */
    }
    fprintf(out, ",%d,%d,%d,%d,%d,%d,%d,%d", (int)summary->resource_capacity[CORE_RES_FOOD],
            (int)summary->population, (int)summary->average_mood, (int)summary->homeless, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            (int)summary->employed, (int)summary->building_count, (int)summary->rank,
            (int)summary->threat_strength);
    fprintf(out, ",%d,%d,%d,%d,%d,%d,%d", (int)summary->weather, (int)summary->nature_event, /* 지정 스트림에 서식 문자열을 기록함 */
            (int)summary->sick_count, (int)summary->cold_houses, (int)summary->merchant_days_left,
            (int)summary->threat_type, (int)summary->guards);
    fprintf(out, ",%d,%d,%d\n", (int)summary->defense, (int)summary->research_done, (int)summary->outcome); /* 지정 스트림에 서식 문자열을 기록함 */
}

static uint32_t soak_random(uint32_t *state) { /* soak 난수 관련 처리를 수행함 */
    uint32_t x = *state; /* 가로좌표(x): 초기값으로 상태(state) 이용 */
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5; /* 가로좌표(x): x << 5 비트를 반전함 */
    *state = x;
    return x; /* 가로좌표(x) 반환 */
}

static int32_t soak_pick(uint32_t *state, int32_t lo, int32_t hi) { /* soak 처리를 선택함 */
    return lo + (int32_t)(soak_random(state) % (uint32_t)(hi - lo + 1)); /* lo + (int32_t)(soak_random(state) % (uint32_t)(hi - lo + 1)) 반환 */
}

static int poke_invalid_calls(CoreWorld *world) { /* poke_invalid_calls 함수의 처리 범위를 정의함 */
    uint8_t tiny[4]; /* tiny[4] 저장 공간을 선언함 */
    uint64_t before = 0;
    uint64_t after = 1;
    int32_t id = 0; /* 식별자(id): 초기값으로 0 이용 */
    int32_t reason = 0;
    int ok = 1;
    (void)core_state_hash(world, &before); /* 현재 월드의 의미 상태 해시를 계산함 */
    ok &= core_tick(world, 0) == CORE_ERR_INVALID_ARG;
    ok &= core_tick(world, -3) == CORE_ERR_INVALID_ARG;
    ok &= core_copy_terrain(world, tiny, (int32_t)sizeof(tiny)) == CORE_ERR_BUFFER_TOO_SMALL; /* 성공여부(ok): core_copy_terrain(world, tiny, (int32_t)sizeof(tiny)) == CORE_ERR_BUFFER_… 공통 비트를 남김 */
    ok &= core_get_summary(world, NULL) == CORE_ERR_NULL_ARG;
    ok &= core_save(world, "") == CORE_ERR_INVALID_ARG;
    ok &= core_place_building(world, CORE_BLD_KEEP, 10, 10, &id, &reason) == CORE_ERR_REJECTED; /* 성공여부(ok): core_place_building(world, CORE_BLD_KEEP, 10, 10, &id, &reason) == CORE_E… 공통 비트를 남김 */
    ok &= core_place_building(world, 999, 10, 10, &id, &reason) == CORE_ERR_REJECTED;
    ok &= core_place_building(world, CORE_BLD_HOUSE, -50, 9999, &id, &reason) == CORE_ERR_REJECTED;
    ok &= core_demolish(world, -1) == CORE_ERR_NOT_FOUND; /* 성공여부(ok): core_demolish(world, -1) == CORE_ERR_NOT_FOUND 공통 비트를 남김 */
    ok &= core_assign_worker(world, 999999, 1) == CORE_ERR_NOT_FOUND;
    ok &= core_villager_arrived(world, 999999, 1) == CORE_ERR_NOT_FOUND;
    ok &= core_set_auto_assign(world, 1, 7) == CORE_ERR_INVALID_ARG; /* 성공여부(ok): core_set_auto_assign(world, 1, 7) == CORE_ERR_INVALID_ARG 공통 비트를 남김 */
    ok &= core_report_building_damage(world, 1, 1, -5) == CORE_ERR_INVALID_ARG;
    ok &= core_report_enemy_killed(world, 99999, 1) == CORE_IGNORED;
    ok &= core_report_raid_ended(world, -1) == CORE_IGNORED; /* 성공여부(ok): core_report_raid_ended(world, -1) == CORE_IGNORED 공통 비트를 남김 */
    ok &= core_report_loot(world, 99999, 1, 1, NULL) == CORE_IGNORED;
    (void)core_state_hash(world, &after);
    return ok && before == after; /* ok && before == after 반환 */
}

static void random_commands(BotContext *bot, uint32_t *random_state) { /* 난수 명령목록 관련 처리를 수행함 */
    CoreVillagerView *views; /* 주민 조회값(views) 저장 공간을 선언함 */
    int32_t villager_count = 0;
    int32_t i;
    int32_t id; /* 식별자(id) 저장 공간을 선언함 */
    int32_t reason;
    int32_t placed;
    if (!refresh_buildings(bot)) { /* !refresh_buildings(bot) 조건에 따라 분기함 */
        return;
    }
    for (i = 0; i < 6; i++) { /* i = 0부터 i < 6 동안 반복함 */
        int32_t type = soak_pick(random_state, 1, CORE_BLD_COUNT - 1);
        int32_t x = bot->summary.keep_x + soak_pick(random_state, -16, 16);
        int32_t y = bot->summary.keep_y + soak_pick(random_state, -16, 16); /* 세로좌표(y): 초기값으로 bot->summary.keep_y + soak_pick(random_state, -16, 16) 이용 */
        (void)core_place_building(bot->world, type, x, y, &id, &reason);
    }
    (void)core_place_line(bot->world, soak_pick(random_state, 0, 1) ? CORE_BLD_ROAD : CORE_BLD_WALL, /* 줄 처리를 배치함 (core_place_line) */
                          bot->summary.keep_x + soak_pick(random_state, -12, 12),
                          bot->summary.keep_y + soak_pick(random_state, -12, 12),
                          bot->summary.keep_x + soak_pick(random_state, -12, 12), /* core_place_line 호출의 후속 인자를 지정함: bot->summary.keep_x + soak_pick(random_state, -12, 12) */
                          bot->summary.keep_y + soak_pick(random_state, -12, 12), &placed, &reason);
    if (bot->building_count > 1 && soak_pick(random_state, 0, 3) == 0) {
        (void)core_demolish(bot->world, /* 철거 처리에 core_demolish 함수를 이용함 */
                            bot->buildings[soak_pick(random_state, 0, bot->building_count - 1)].id);
    }
    (void)core_remove_road(bot->world, bot->summary.keep_x + soak_pick(random_state, -12, 12), /* 도로 처리를 제거함 (core_remove_road) */
                           bot->summary.keep_y + soak_pick(random_state, -12, 12));
    views =
        (CoreVillagerView *)malloc((size_t)(bot->summary.villager_count_hint + 1) * sizeof(CoreVillagerView)); /* views의 초기값·계산식을 이어 구성함 */
    if (views != NULL &&
        core_copy_villagers(bot->world, views, bot->summary.villager_count_hint + 1, &villager_count) ==
            CORE_OK && /* core_copy_villagers 호출의 후속 인자를 지정함: CORE_OK && */
        villager_count > 0 && bot->building_count > 0) {
        const CoreVillagerView *v = &views[soak_pick(random_state, 0, villager_count - 1)];
        int32_t target = bot->buildings[soak_pick(random_state, 0, bot->building_count - 1)].id; /* 목표(target): 초기값으로 bot->buildings[soak_pick(random_state, 0, bot->building_count - 1)].id 이용 */
        int32_t gold;
        (void)core_trade(bot->world, soak_pick(random_state, 0, CORE_RES_COUNT - 1),
                         soak_pick(random_state, 0, 1) ? soak_pick(random_state, 1, 4) /* soak 처리를 선택함 (soak_pick) */
                                                       : -soak_pick(random_state, 1, 4),
                         &gold, &reason);
        (void)core_merchant_accept(bot->world, soak_pick(random_state, 0, CORE_MERCHANT_MAX_DEALS - 1), /* 상인 accept 처리에 core_merchant_accept 함수를 이용함 */
                                   &reason);
        (void)core_repair(bot->world, target, &reason);
        (void)core_start_research(bot->world, soak_pick(random_state, -2, CORE_MAX_RESEARCH + 2), &reason); /* 연구 처리를 시작함 (core_start_research) */
        (void)core_rank_up(bot->world, &reason);
        switch (soak_pick(random_state, 0, 4)) {
        case 0: /* 0인 경우를 처리함 */
            (void)core_assign_worker(bot->world, v->id, target);
            break;
        case 1: /* 1인 경우를 처리함 */
            (void)core_unassign_worker(bot->world, v->id);
            break;
        case 2: /* 2인 경우를 처리함 */
            (void)core_release_worker(bot->world, v->id);
            break;
        case 3: /* 3인 경우를 처리함 */
            (void)core_villager_arrived(bot->world, v->id, v->intent_rev - 1); /* 오래된 보고 */
            break;
        default:
            (void)core_villager_unreachable(bot->world, v->id, v->intent_rev); /* 주민 unreachable 처리에 core_villager_unreachable 함수를 이용함 */
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    free(views); /* 주민 조회값(views)의 동적 메모리를 해제함 */
}

static double now_ms(void) { /* now_ms 함수의 처리 범위를 정의함 */
#if defined(TIME_UTC) /* #if defined(TIME_UTC) 전처리 조건으로 구현을 선택함 */
    struct timespec ts;
    if (timespec_get(&ts, TIME_UTC) != 0) {
        return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0; /* (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0 반환 */
    }
#endif
    return (double)clock() * 1000.0 / CLOCKS_PER_SEC; /* (double)clock() * 1000.0 / CLOCKS_PER_SEC 반환 */
}

int sim_bot_exists(const char *name) { /* sim_bot_exists 함수의 처리 범위를 정의함 */
    return name && (!strcmp(name, "idle") || !strcmp(name, "reasonable")); /* name && (!strcmp(name, "idle") || !strcmp(name, "reasonable")) 반환 */
}
int sim_bot_daily(CoreWorld *world, const char *name) { /* sim bot 처리를 하루 처리를 수행함 */
    if (!world || !sim_bot_exists(name)) /* !world || !sim_bot_exists(name) 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    return strcmp(name, "idle") ? sim_expansion_bot_daily(world) : CORE_OK; /* strcmp(name, "idle") ? sim_expansion_bot_daily(world) : CORE_OK 반환 */
}
void sim_print_bots(void) { printf("idle, reasonable\n"); } /* sim_print_bots 함수의 처리 범위를 정의함 */
static GameSession *open_session(const CoreDefs *defs, int seed, int difficulty, const char *name) { /* 열기 게임세션 관련 처리를 수행함 */
    GameSession *s = (GameSession *)calloc(1, sizeof(*s));
    if (!s)
        return NULL; /* 널 포인터 반환 */
    if (game_session_init_shared(s, defs) != CORE_OK ||
        game_session_new(s, name, seed, difficulty) != CORE_OK) {
        game_session_free(s); /* 세션 소유 객체와 월드를 해제함 */
        free(s);
        return NULL; /* 널 포인터 반환 */
    }
    return s; /* 게임 세션(s) 반환 */
}
static void close_session(GameSession *s) { /* 닫기 게임세션 관련 처리를 수행함 */
    if (s) { /* s 조건에 따라 분기함 */
        game_session_free(s);
        free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
    }
}
static int session_tick(GameSession *s) { return game_session_step(s, 1440.0f / s->config.ticks_per_day); } /* session_tick: 경과 시간 진행 결과 반환 */
static void print_csv_header(FILE *out) { /* print_csv_header 함수의 처리 범위를 정의함 */
    fprintf(
        out, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        "day,year,season,gold,mana,food,wood,stone,herbs,logs,clay,bricks,iron_ore,coal,iron,gold_ore,gold_"
        "bar,leather,capacity,population,mood,homeless,employed,buildings,rank,threat_strength,weather,"
        "nature_event,sick,cold_houses,merchant,threat_type,guards,defense,research_done,outcome\n"); /* 순서에 맞춰 "nature_event,sick,cold_houses,merchant,threat_type,guards,defense,research_done,out… 초기 데이터를 배치함 */
}
int sim_run_simulation(int days, int32_t seed, int difficulty, const char *bot_name, const char *csv_path, /* sim run 시뮬레이션 관련 처리를 수행함 */
                       const CoreDefs *defs, int print_events) { /* sim_run_simulation 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    GameSession *s;
    FILE *out = stdout;
    int day, tick, status = 0; /* int day, tick, status: 0 저장 */
    if (!sim_bot_exists(bot_name))
        return 1;
    s = open_session(defs, seed, difficulty, "Simulation"); /* 게임 세션(s): open_session 반환값 저장 */
    if (!s)
        return 1;
    if (csv_path) { /* csv_path 조건에 따라 분기함 */
        out = platform_fopen_utf8(csv_path, "wb");
        if (!out) {
            close_session(s); /* 닫기 게임세션 처리에 close_session 함수를 이용함 */
            return 1; /* 1 반환 */
        }
    }
    print_csv_header(out); /* print_csv_header 함수를 호출함 */
    write_csv_row(out, &s->summary);
    for (day = 0; day < days && !status && s->summary.outcome != CORE_OUTCOME_LOST; day++) {
        if (sim_bot_daily(s->world, bot_name) != CORE_OK) { /* sim_bot_daily(s->world, bot_name) != CORE_OK 조건에 따라 분기함 */
            status = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        for (tick = 0; tick < s->config.ticks_per_day; tick++) {
            CoreEventView event; /* 사건(event) 저장 공간을 선언함 */
            int rc;
            if (strcmp(bot_name, "idle") && s->summary.minute_of_day == 720)
                sim_expansion_bot_trade(s->world); /* sim 확장규칙 bot 거래 처리에 sim_expansion_bot_trade 함수를 이용함 */
            rc = session_tick(s);
            if (rc == CORE_ERR_REJECTED && s->summary.outcome == CORE_OUTCOME_LOST)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            if (rc != CORE_OK || core_validate(s->world)) {
                status = 1;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
            while (core_poll_event(s->world, &event) == 1)
                if (print_events && event.type != CORE_EVT_PRODUCED) { /* print_events && event.type != CORE_EVT_PRODUCED 조건에 따라 분기함 */
                    char text[256];
                    fmt_event(&event, text, sizeof(text));
                    fprintf(stderr, "[%d] %s\n", s->summary.day, text); /* 지정 스트림에 서식 문자열을 기록함 */
                }
        }
        write_csv_row(out, &s->summary); /* csv 행 처리를 기록함 (write_csv_row) */
    }
    if (out != stdout && fclose(out))
        status = 1; /* 처리상태(status): 1 저장 */
    printf(u8"시뮬레이션 종료: %d일, 주민 %d명, 등급 %s, 오류 %d\n", s->summary.day, s->summary.population,
           fmt_rank_name(s->summary.rank), status);
    close_session(s); /* 닫기 게임세션 처리에 close_session 함수를 이용함 */
    return status;
}
static int session_roundtrip(GameSession *s, const char *path) { /* 게임세션 roundtrip 관련 처리를 수행함 */
    uint64_t before = 0, after = 1;
    int rc = game_session_checkpoint(s, 0);
    if (rc == CORE_OK) /* rc == CORE_OK 조건에 따라 분기함 */
        rc = core_save(s->world, path);
    if (rc == CORE_ERR_REJECTED)
        return 1; /* 1 반환 */
    if (rc != CORE_OK || core_state_hash(s->world, &before) != CORE_OK)
        return 0;
    if (game_session_load(s, path, NULL) != CORE_OK || core_state_hash(s->world, &after) != CORE_OK) /* game_session_load(s, path, NULL) != CORE_OK || core_state_hash(s->world, &after) != CORE_OK 조건에 따라 분기함 */
        return 0;
    return before == after && !core_validate(s->world); /* before == after && !core_validate(s->world) 반환 */
}
static int soak_one_seed(int days, int32_t seed, const CoreDefs *defs, long *ticks_run) { /* soak one 시드 관련 처리를 수행함 */
    GameSession *s = open_session(defs, seed, seed % CORE_DIFF_COUNT, "Soak"); /* 게임 세션(s): 초기값으로 open_session 반환값 이용 */
    BotContext bot = {0};
    uint32_t random_state = (uint32_t)seed * 2654435761u + 1u;
    long done, budget = (long)days * 144; /* long done, budget: (long)days * 144 저장 */
    int failures = 0, restarts = 0, last_day;
    char path[80], backup[88];
    if (!s) /* 게임 세션(s) 중 0 또는 널인 값이 있는지 확인함 */
        return 1;
    snprintf(path, sizeof(path), "soak_%d.sav", (int)seed);
    snprintf(backup, sizeof(backup), "%s.bak", path); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    last_day = s->summary.day;
    for (done = 0; done < budget && !failures;) {
        uint32_t roll = soak_random(&random_state); /* roll: 초기값으로 soak_random 반환값 이용 */
        int rc;
        if (s->summary.outcome == CORE_OUTCOME_LOST) {
            if (!session_roundtrip(s, path)) { /* !session_roundtrip(s, path) 조건에 따라 분기함 */
                failures++;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
            restarts++;
            if (game_session_new(s, "Soak", seed + 100000 * restarts, seed % CORE_DIFF_COUNT) != CORE_OK) { /* game_session_new(s, "Soak", seed + 100000 * restarts, seed % CORE_DIFF_COUNT) != CORE_OK 조건에 따라 분기함 */
                failures++;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
            last_day = s->summary.day; /* 마지막값 일(last_day): s->summary.day 저장 */
        }
        rc = session_tick(s);
        if (rc != CORE_OK || core_validate(s->world)) { /* rc != CORE_OK || core_validate(s->world) 조건에 따라 분기함 */
            failures++;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        done++; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
        (*ticks_run)++;
        if (last_day != s->summary.day) {
            last_day = s->summary.day; /* 마지막값 일(last_day): s->summary.day 저장 */
            bot.world = s->world;
            if (roll % 3)
                sim_bot_daily(s->world, "reasonable"); /* sim bot 처리를 하루 처리를 수행함 (sim_bot_daily) */
            else
                random_commands(&bot, &random_state);
            if (roll % 10 == 0 && !session_roundtrip(s, path)) /* roll % 10 == 0 && !session_roundtrip(s, path) 조건에 따라 분기함 */
                failures++;
            if (roll % 13 == 0 && !poke_invalid_calls(s->world))
                failures++; /* failures를 1 증가시킴 */
        }
        if (roll % 7 == 0) {
            CoreEventView event; /* 사건(event) 저장 공간을 선언함 */
            while (core_poll_event(s->world, &event) == 1) { /* core_poll_event(s->world, &event) == 1인 동안 반복함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    if (failures)
        fprintf(stderr, "soak seed=%d tick=%ld day=%d error=%d\n", seed, done, s->summary.day, s->last_error);
    free(bot.buildings); /* bot의 건물 조회값(buildings)의 동적 메모리를 해제함 */
    close_session(s);
    remove(path);
    remove(backup); /* 지정 경로의 파일을 제거함 */
    return failures;
}
int sim_run_soak(int days, int seeds, int32_t first_seed, const CoreDefs *defs) { /* sim_run_soak 함수의 처리 범위를 정의함 */
    int i;
    int failed_seeds = 0;
    long ticks_run = 0; /* 틱수 run(ticks_run): 초기값으로 0 이용 */
    for (i = 0; i < seeds; i++) {
        int32_t seed = first_seed + i;
        if (soak_one_seed(days, seed, defs, &ticks_run) != 0) { /* soak_one_seed(days, seed, defs, &ticks_run) != 0 조건에 따라 분기함 */
            failed_seeds++; /* failed_seeds를 1 증가시킴 */
        }
    }
    if (failed_seeds == 0) { /* failed_seeds == 0 조건에 따라 분기함 */
        printf(u8"소크 테스트 통과: 시드 %d개 × %d일, 틱 %ld번, 불변 조건 위반 0\n", seeds, days, ticks_run);
        return 0; /* 0 반환 */
    }
    printf(u8"소크 테스트 실패: 시드 %d개 중 %d개에서 문제\n", seeds, failed_seeds);
    return 1; /* 1 반환 */
}
int sim_run_bench(int villagers, int enemies, int32_t seed, const CoreDefs *defs) { /* sim_run_bench 함수의 처리 범위를 정의함 */
    GameSession *s = open_session(defs, seed, CORE_DIFF_NORMAL, "Bench"); /* 게임 세션(s): 초기값으로 open_session 반환값 이용 */
    double total = 0, slowest = 0;
    int tick, measured = 0, rc = CORE_OK;
    if (!s) /* 게임 세션(s) 중 0 또는 널인 값이 있는지 확인함 */
        return 1;
    rc = core_debug_stress(s->world, villagers, enemies);
    if (rc == CORE_OK) /* rc == CORE_OK 조건에 따라 분기함 */
        rc = game_session_refresh(s);
    for (tick = 0; rc == CORE_OK && tick < s->config.ticks_per_day * 6; tick++) {
        double start = now_ms(), spent; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
        rc = session_tick(s);
        spent = now_ms() - start;
        if (tick >= s->config.ticks_per_day) { /* tick >= s->config.ticks_per_day 조건에 따라 분기함 */
            total += spent;
            if (spent > slowest)
                slowest = spent; /* slowest: spent 저장 */
            measured++; /* measured를 1 증가시킴 */
        }
    }
    printf(u8"공용 이동·전투 포함: %d틱 평균 %.3f ms 최대 %.3f ms, 오류 %d\n", measured, /* 콘솔에 서식 문자열을 출력함 */
           measured ? total / measured : 0, slowest, rc);
    close_session(s);
    return rc != CORE_OK; /* rc != CORE_OK 반환 */
}
